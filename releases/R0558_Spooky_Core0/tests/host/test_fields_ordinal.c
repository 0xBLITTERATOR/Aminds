/*
 * test_fields_ordinal.c - R0558 (ADR-0085 Amendment A3 S1 (b), RATIFIED 2026-11-14): THE ORDINAL CONVENTION OF `tmaxf`. The stage passes `watch.fields` (= bus.fields_closed, am_machine.c
 * :1479-1493; incremented only at am_bus.c:124) to board_cores_k_field_end. This test runs the real machine (a zero ROM: the CPU executes whatever it finds, the beam runs) and
 * checks the convention A3 states: after the k-th display frame callback fields_closed is k - the 1-based ordinal of the field that closed, the same count as a harness that
 * counts completed fields (r0558_prof.c's `field`) - and that it advances by exactly one per field. (A /KBRST rewinds timing.frame, which the status line's frame= prints, and
 * not fields_closed: am_machine.c:1479-1493, cited; the reader maps tmaxf to the harness's field counter, not to frame=.)
 */
#include <stdio.h>
#include <string.h>
#include "aminds/am_machine.h"
#include "aminds/am_memory.h"
#include "aminds/am_display_sink.h"
static am_machine_t m; static uint8_t rom[262144]; static unsigned frames;
static void on_line(void *c, const am_display_line_t *l) { (void)c; (void)l; }
static void on_frame(void *c) { (void)c; frames++; }
int main(void)
{
    am_display_sink_t ds; unsigned long steps = 0; unsigned last = 0, bad = 0, seen = 0;
    printf("=== R0558 test_fields_ordinal: fields_closed after the k-th frame is k (tmaxf's ordinal) ===\n");
    if (am_machine_init(&m) != AM_OK || am_memory_load_rom(&m.memory, rom, sizeof rom) != AM_OK || am_machine_reset(&m) != AM_OK) { printf("  [FAIL] machine setup\n"); return 1; }
    memset(&ds, 0, sizeof ds); ds.on_line = on_line; ds.on_frame = on_frame;
    if (am_machine_attach_display_sink(&m, &ds) != AM_OK) { printf("  [FAIL] sink\n"); return 1; }
    while (frames < 6 && steps < 80000000ul) {
        (void)am_machine_step(&m); steps++;
        if (frames != last) { seen++; if (m.bus.fields_closed != (uint64_t)frames) bad++; last = frames; }
    }
    printf("  [%s] fields_closed equals the frame count after each of %u frames (%u mismatches)\n", (bad == 0 && seen >= 6) ? "PASS" : "FAIL", seen, bad);
    return (bad == 0 && seen >= 6) ? 0 : 1;
}
