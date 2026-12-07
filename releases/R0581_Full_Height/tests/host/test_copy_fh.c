/* test_copy_fh.c - R0581 Gate 3 (ADR-0058 A6.D8, RATIFIED by Francesco 2026-12-06, "a: ratifico; Q-1 (b) alleggerisci; Q-2 compila (Recommended)";
 * ADR-0072 A1.D3 annotated; specs/full_height.txt revision 3, section 3, T-TCOPY; FH-4.1 .. FH-4.3): the presentation log ACCEPTS the tall frame's declared
 * copy range (29, 284, 0, 908) - one contiguous range a row, the whole line, lines 29..312 - and REFUSES (29, 284, 0, 913), a range that leaves its slot
 * (first + periods > 912); the 512 frames' ranges (44, 257, 0, 908) and (44, 256, 258, 640) are accepted as today. Model in force: Opus 5.5. R0579's
 * test_copy_va.c shape (the machine is unchanged: FH-I.1). */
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
    printf("=== R0581 test_copy_fh (T-TCOPY, the range) ===\n");
    memset(ROM, 0, sizeof ROM); rom_parked(ROM);
    memset(&M, 0, sizeof M);
    if (am_machine_init(&M) != AM_OK || am_memory_load_rom(&M.memory, ROM, (uint32_t)sizeof ROM) != AM_OK || am_machine_reset(&M) != AM_OK) { printf("  [FAIL] setup\n"); return 1; }
    ds.on_line = nop_line; ds.on_frame = nop_frame; ds.ctx = NULL;
    if (am_machine_attach_display_sink(&M, &ds) != AM_OK || am_machine_present_start(&M, &L) != AM_OK) { printf("  [FAIL] setup (sink, log)\n"); return 1; }
    CHECK(am_machine_present_window(&M, 29u, 284u, 0u, 913u) == AM_ERROR_INVALID_ARGUMENT, "(29, 284, 0, 913): 0 + 913 > 912 is REFUSED");
    CHECK(am_machine_present_window(&M, 29u, 284u, 0u, 908u) == AM_OK, "(29, 284, 0, 908): the tall frame's range is accepted");
    CHECK(L.win_line0 == 29u && L.win_lines == 284u && L.win_per0 == 0u && L.win_pers == 908u, "the log stores 29, 284, 0, 908 (lines 29..312, periods 0..907)");
    CHECK(am_machine_present_window(&M, 44u, 257u, 0u, 908u) == AM_OK, "(44, 257, 0, 908): the WIDE and MID 512 rungs' range is accepted (as today)");
    CHECK(am_machine_present_window(&M, 44u, 256u, 258u, 640u) == AM_OK, "(44, 256, 258, 640): the STD rung's range is accepted (as today)");
    printf("test_copy_fh: %s\n", fails ? "FAILURES" : "every case as declared");
    return fails ? 1 : 0;
}
