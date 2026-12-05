/* test_copy_range_refusal.c - R0550 Gate 3 (specs/presented_area.md 2, T-COPY): the presentation log refuses a copy range that leaves its slot
 * (first + periods > 912), which is WHY the declared range is the rectangle CLIPPED to the slot (242, 670), not (242, 672); and accepts (242, 670),
 * the board's range at margin 16, and (258, 640), the fallback's. Model in force: Sonnet 5.5. R0532's T-WIN is the setter's own test.
 * R0579: A5 replaced this rule (ADR-0058 Amendment A5, RATIFIED by Francesco 2026-12-04, "a: ratifico (Recommended)"; A5.D8, ADR-0072 A1.D3 annotated;
 * R0579 specs/visible_area.txt 4, VA-4.1): a rung with a tail (margin 16 is A5's MID rung, tail 6) reads row v+1's periods 0..5, so its declared range is
 * (0, 908) over 257 lines, not (242, 670) over 256; the log's refusal of a range that leaves the slot is unchanged. Amended in place; no new case. */
#include <stdio.h>
#include <string.h>
#include "aminds/am_machine.h"
#include "aminds/am_present.h"
#include "aminds/am_display_sink.h"
#include "../../../R0528_Presentation/tests/host/synth_rom.h"
static am_machine_t M; static am_present_log_t L; static unsigned char ROM[262144];
static void nop_line(void *c, const am_display_line_t *l) { (void)c; (void)l; }
static void nop_frame(void *c) { (void)c; }
static int fails;
#define CHECK(c, ...) do { if (c) { printf("  [PASS] "); } else { printf("  [FAIL] "); fails++; } printf(__VA_ARGS__); printf("\n"); } while (0)
int main(void)
{
    am_display_sink_t ds;
    printf("=== R0550 test_copy_range_refusal (T-COPY, the clip) ===\n");
    memset(ROM, 0, sizeof ROM); rom_parked(ROM);
    memset(&M, 0, sizeof M);
    if (am_machine_init(&M) != AM_OK || am_memory_load_rom(&M.memory, ROM, (uint32_t)sizeof ROM) != AM_OK || am_machine_reset(&M) != AM_OK) { printf("  [FAIL] setup\n"); return 1; }
    ds.on_line = nop_line; ds.on_frame = nop_frame; ds.ctx = NULL;
    if (am_machine_attach_display_sink(&M, &ds) != AM_OK || am_machine_present_start(&M, &L) != AM_OK) { printf("  [FAIL] setup (sink, log)\n"); return 1; }
    CHECK(am_machine_present_window(&M, 44u, 256u, 242u, 672u) == AM_ERROR_INVALID_ARGUMENT, "first 242 + periods 672 = 914 > 912 is REFUSED (the rectangle's end exceeds the slot by 2)");
    /* R0579: A5 replaced this rule - the board's range at margin 16 is (0, 908) over 257 lines (A5.D8) */
    CHECK(am_machine_present_window(&M, 44u, 257u, 0u, 908u) == AM_OK, "(44, 257, 0, 908), 0 + 908 <= 912, is accepted: the board's range at margin 16 (R0579: A5 replaced this rule)");
    CHECK(L.win_line0 == 44u && L.win_lines == 257u && L.win_per0 == 0u && L.win_pers == 908u, "the log stores 44, 257, 0 and 908 (R0579: A5 replaced this rule)");
    CHECK(am_machine_present_window(&M, 44u, 256u, 258u, 640u) == AM_OK, "(258, 640), the fallback's range, is accepted");
    printf("test_copy_range_refusal: %s\n", fails ? "FAILURES" : "every case as declared");
    return fails ? 1 : 0;
}
