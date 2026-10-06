/* Gate 2 reviewer's measurement (scratch, not part of the repository): on HEAD's in-clock machine,
 * how many steps cross a field wrap and then deliver window rows (vpos 44..299) of the new field
 * before the step ends (ADR-0072 D8 (ii)); how many cross two wraps; does lace/lof at on_frame
 * equal lace/lof at the step's end. */
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "aminds/am_machine.h"
#include "aminds/am_disk_medium.h"
#include "aminds/am_display_sink.h"
static am_machine_t m; static am_disk_medium_t med; static unsigned char rom[262144];
static unsigned fr_in_step, win_after, lace_at, lof_at;
static uint64_t frames, steps_wrap, steps_2wrap, steps_win_after, rows_win_after, par_mismatch, maxwin_after;
static void ol(void *c, const am_display_line_t *l) { (void)c; if (fr_in_step && l->vpos >= 44u && l->vpos < 300u && l->units) win_after++; }
static void of(void *c) { (void)c; fr_in_step++; frames++; lace_at = m.timing.lace & 1u; lof_at = m.timing.lof & 1u; }
int main(int argc, char **argv)
{
    FILE *f; am_display_sink_t s; uint64_t nf, steps = 0;
    if (argc < 4) return 2;
    f = fopen(argv[1], "rb"); if (!f || fread(rom, 1, sizeof rom, f) != sizeof rom) return 2; fclose(f);
    f = fopen(argv[2], "rb"); if (!f || fread(med.bytes, 1, sizeof med.bytes, f) != sizeof med.bytes) return 2; fclose(f);
    nf = strtoull(argv[3], 0, 10);
    if (am_machine_init(&m) != AM_OK || am_memory_load_rom(&m.memory, rom, sizeof rom) != AM_OK || am_machine_reset(&m) != AM_OK || am_machine_disk_insert(&m, &med) != AM_OK) return 3;
    s.on_line = ol; s.on_frame = of; s.ctx = 0; if (am_machine_attach_display_sink(&m, &s) != AM_OK) return 3;
    while (frames < nf) {
        fr_in_step = 0; win_after = 0;
        if (am_machine_step(&m) != AM_OK) { fprintf(stderr, "step failed\n"); return 4; }
        steps++;
        if (fr_in_step) {
            steps_wrap++; if (fr_in_step >= 2) steps_2wrap++;
            if (win_after) { steps_win_after++; rows_win_after += win_after; if (win_after > maxwin_after) maxwin_after = win_after; }
            if ((m.timing.lace & 1u) != lace_at || (m.timing.lof & 1u) != lof_at) par_mismatch++;
        }
    }
    printf("frames=%llu steps=%llu wrap_steps=%llu two_wrap_steps=%llu steps_with_window_rows_after_wrap=%llu rows=%llu max_rows_in_one_step=%llu parity_at_wrap_vs_step_end_mismatch=%llu\n",
        (unsigned long long)frames, (unsigned long long)steps, (unsigned long long)steps_wrap, (unsigned long long)steps_2wrap,
        (unsigned long long)steps_win_after, (unsigned long long)rows_win_after, (unsigned long long)maxwin_after, (unsigned long long)par_mismatch);
    return 0;
}
