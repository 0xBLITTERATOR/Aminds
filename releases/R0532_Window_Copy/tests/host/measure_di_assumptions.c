/* R0532 A2 Gate 3, spec r3 section 2 item 6 (m-d): the two [inferred] assumptions behind dI_s, MEASURED on the host machine.
 *
 *   (1) every line produces exactly one Denise row: rows_produced (src/machine/am_denise.c:2173, include/aminds/am_denise.h:115)
 *       against fields x 312 (LACE clear), and - stronger - the number of lines the sink receives between two field markers;
 *   [R0550 (ADR-0058 A3): production now declares (242, 670), the rectangle clipped to the slot; Gate 0 measured 908 `units` on every row; this assumption (2) is the mechanism's own and is unchanged.]
 *   (2) every windowed row (vpos 44 .. 299, the declared lines) has units >= 898, so that the log's copy takes the full 640
 *       periods (first period 258: 258 + 640 = 898; src/machine/am_bus.c:1418-1439): the minimum `units` over those rows.
 *
 * The run is the one T-PICT-W makes of State of the Art (the machine with a presentation log, the board's window declared, every
 * step draining), without the framebuffer: the sink counts lines. Reports over all fields and over the steady state of the
 * sitting (machine time >= 65 s, i.e. from field index 3,250 at 50 fields a second); both are printed because a clean boot-time
 * outlier is not a failure of the steady state and a steady-state one would be.
 *   usage: measure_di_assumptions <rom> <adf> <fields>      exit 0 always when the run completed; the verdicts are printed (PASS/FAIL lines).
 * Built against the tree under test: -I<tree>/include <tree>'s libaminds_machine.a. */
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "aminds/am_machine.h"
#include "aminds/am_disk_medium.h"
#include "aminds/am_display_sink.h"
#include "aminds/am_present.h"
#include "aminds/am_chipset.h"
static am_machine_t m;
static am_disk_medium_t med;
static unsigned char rom[262144];
static am_present_log_t plog;
static uint64_t lines_total, lines_this_field, win_rows, win_rows_short_all, win_rows_short_steady, nonwin_rows;
static unsigned min_units_all = 0xFFFFu, min_units_steady = 0xFFFFu;
static uint64_t fields_seen, bad_field_lines, lace_fields;
static unsigned steady_from;   /* first field index of the steady state */
static unsigned first_bad_field_line = 0, hist312;
static void on_line(void *ctx, const am_display_line_t *l)
{
    (void)ctx;
    lines_total++; lines_this_field++;
    if (l->vpos >= AM_CHIPSET_PAL_STD_WINDOW_FIRST_LINE &&
        (unsigned)l->vpos < AM_CHIPSET_PAL_STD_WINDOW_FIRST_LINE + AM_CHIPSET_PAL_STD_WINDOW_LINES) {
        win_rows++;
        if (l->units < min_units_all) min_units_all = l->units;
        if (l->units < 898u) win_rows_short_all++;
        if (fields_seen >= steady_from) {
            if (l->units < min_units_steady) min_units_steady = l->units;
            if (l->units < 898u) win_rows_short_steady++;
        }
    } else nonwin_rows++;
}
static void on_frame(void *ctx)
{
    (void)ctx;
    if (lines_this_field != 312u) {
        bad_field_lines++;
        if (!first_bad_field_line) first_bad_field_line = (unsigned)lines_this_field;
    } else hist312++;
    lines_this_field = 0u;
}
int main(int argc, char **argv)
{
    FILE *f; am_display_sink_t sink; am_line_watch_t watch; uint32_t nfields, done = 0;
    if (argc < 4) return 2;
    f = fopen(argv[1], "rb"); if (!f || fread(rom, 1, sizeof rom, f) != sizeof rom) return 2; fclose(f);
    f = fopen(argv[2], "rb"); if (!f || fread(med.bytes, 1, sizeof med.bytes, f) != sizeof med.bytes) return 2; fclose(f);
    nfields = (uint32_t)atol(argv[3]);
    steady_from = 3250u;
    if (am_machine_init(&m) != AM_OK || am_memory_load_rom(&m.memory, rom, (uint32_t)sizeof rom) != AM_OK ||
        am_machine_reset(&m) != AM_OK || am_machine_disk_insert(&m, &med) != AM_OK) return 3;
    memset(&sink, 0, sizeof sink); sink.on_line = on_line; sink.on_frame = on_frame;
    if (am_machine_attach_display_sink(&m, &sink) != AM_OK) return 3;
    if (am_machine_present_start(&m, &plog) != AM_OK) return 3;
    if (am_machine_present_window(&m, AM_CHIPSET_PAL_STD_WINDOW_FIRST_LINE, AM_CHIPSET_PAL_STD_WINDOW_LINES,
                                  AM_CHIPSET_PAL_STD_WINDOW_FIRST_PERIOD, AM_CHIPSET_PAL_STD_WINDOW_PERIODS) != AM_OK) return 3;
    am_line_watch_init(&watch, &m);
    while (done < nfields) {
        unsigned b;
        if (am_machine_step(&m) != AM_OK) { fprintf(stderr, "step failed\n"); return 4; }
        b = am_line_watch_step(&watch, &m);
        if (b & AM_LINE_WATCH_FIELD) { done++; fields_seen = done; if (m.timing.lace) lace_fields++; }
    }
    printf("fields=%u frame_counter=%llu rows_produced=%llu rows_dropped=%llu sink_lines=%llu (fields x 312 = %llu)\n", done,
           (unsigned long long)m.timing.frame, (unsigned long long)m.denise.rows_produced, (unsigned long long)m.denise.rows_dropped,
           (unsigned long long)lines_total, (unsigned long long)done * 312ull);
    printf("fields whose sink line count between markers is 312: %u of %llu; not 312: %llu (first odd count %u); fields with LACE set at the hook: %llu\n",
           hist312, (unsigned long long)(hist312 + bad_field_lines), (unsigned long long)bad_field_lines, first_bad_field_line, (unsigned long long)lace_fields);
    printf("window rows (vpos %d..%d): %llu; min units over all fields %u (rows with units < 898: %llu); steady state (field index >= %u): min units %u (rows < 898: %llu)\n",
           AM_CHIPSET_PAL_STD_WINDOW_FIRST_LINE, AM_CHIPSET_PAL_STD_WINDOW_FIRST_LINE + AM_CHIPSET_PAL_STD_WINDOW_LINES - 1,
           (unsigned long long)win_rows, min_units_all, (unsigned long long)win_rows_short_all, steady_from, min_units_steady, (unsigned long long)win_rows_short_steady);
    printf("%s assumption 1 (one Denise row per line): rows_produced - fields x 312 = %lld; every field has 312 sink lines: %s\n",
           (bad_field_lines == 0 && m.denise.rows_dropped == 0) ? "[PASS]" : "[FAIL]",
           (long long)m.denise.rows_produced - (long long)done * 312ll, bad_field_lines == 0 ? "yes" : "no");
    printf("%s assumption 2 (units >= 898 on every windowed row, steady state): min %u\n", (min_units_steady >= 898u) ? "[PASS]" : "[FAIL]", min_units_steady);
    printf("%s assumption 2 over ALL fields (boot included): min %u\n", (min_units_all >= 898u) ? "[PASS]" : "[INFO: boot-time rows shorter]", min_units_all);
    return 0;
}
