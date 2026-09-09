/*
 * denise_trace.c - RESEARCH S2 oracle (research/Denise_Cost, cycle 2).
 *
 * Runs a guest inside am_machine_t exactly as am68k_timed_check does and
 * prints a trace of everything Denise PUBLISHES or a program can OBSERVE:
 *
 *   L <cck> <vpos> <units> <hash>   one line per completed display line -
 *                                   FNV-1a over colour[], code[], sprites[]
 *                                   (the published Display Representation)
 *   S <step> <cck> <clxdat> <hash>  every 997 steps: CLXDAT read through the
 *                                   read-and-clear path (in the deferred
 *                                   build this is a flush point, as it would
 *                                   be for a program), then FNV-1a over the
 *                                   whole Denise + sprite-converter state.
 *
 * Built twice - against the library compiled WITHOUT and WITH
 * AM_RESEARCH_DENISE_DEFER - and the two traces diffed: identical traces on
 * the busy, busy_real and rulez guests are the spike's exactness evidence
 * for the deferred Denise (every published line and every observable
 * register identical, the internal state identical at every sample). The
 * 997-step sampling is deliberately sparse so that most lines run deferred
 * in long batches; a dense sample would flush every step and prove nothing
 * about the batched path.
 */
#include "aminds/am_machine.h"
#include "aminds/am_memory.h"
#include "aminds/am_chipset.h"
#include "aminds/am_timing.h"
#include <stdio.h>
#include <stdlib.h>
#include <stdint.h>
#include <string.h>

#define BOOT_SSP         0x00078000u
#define LOAD_ADDRESS     0x00000FFCu
#define ENTRY_ADDRESS    0x00001000u
#define SAMPLE_EVERY     997ull

static am_machine_t g_machine;

static uint64_t fnv(uint64_t h, const void *p, size_t n)
{
    const unsigned char *b = (const unsigned char *)p;
    size_t i;
    for (i = 0; i < n; i++) {
        h ^= b[i];
        h *= 0x100000001B3ull;
    }
    return h;
}

static uint64_t hash_line(const am_display_line_t *l)
{
    uint64_t h = 0xCBF29CE484222325ull;
    h = fnv(h, l->colour, (size_t)l->units * sizeof(uint16_t));
    h = fnv(h, l->code, (size_t)l->units);
    h = fnv(h, l->sprites, (size_t)l->units);
    h = fnv(h, &l->units, sizeof(l->units));
    h = fnv(h, &l->vpos, sizeof(l->vpos));
    return h;
}

static uint64_t hash_state(const am_chipset_t *c)
{
    uint64_t h = 0xCBF29CE484222325ull;
    h = fnv(h, c->den_sr, sizeof(c->den_sr));
    h = fnv(h, &c->den_sr_left, sizeof(c->den_sr_left));
    h = fnv(h, &c->den_out, sizeof(c->den_out));
    h = fnv(h, c->den_hist, sizeof(c->den_hist));
    h = fnv(h, &c->den_hold, sizeof(c->den_hold));
    h = fnv(h, &c->den_units, sizeof(c->den_units));
    h = fnv(h, &c->den_cur, sizeof(c->den_cur));
    h = fnv(h, &c->den_pf_quiet, sizeof(c->den_pf_quiet));
    h = fnv(h, &c->den_spr_quiet, sizeof(c->den_spr_quiet));
    h = fnv(h, &c->clxdat, sizeof(c->clxdat));
    h = fnv(h, c->spr_sr_a, sizeof(c->spr_sr_a));
    h = fnv(h, c->spr_sr_b, sizeof(c->spr_sr_b));
    h = fnv(h, c->spr_sr_left, sizeof(c->spr_sr_left));
    h = fnv(h, c->spr_out, sizeof(c->spr_out));
    h = fnv(h, c->spr_armed, sizeof(c->spr_armed));
    return h;
}

int main(int argc, char **argv)
{
    am_machine_t *m = &g_machine;
    unsigned char vector_image[8];
    FILE *f;
    uint32_t address = LOAD_ADDRESS;
    unsigned long long steps = 0, max_steps, lines = 0, samples = 0;
    uint16_t last_vpos;
    int byte;

    if (argc != 3) {
        fprintf(stderr, "usage: %s <guest.bin> <steps>\n", argv[0]);
        return 4;
    }
    max_steps = strtoull(argv[2], NULL, 10);
    if (am_machine_init(m) != AM_OK) { fprintf(stderr, "init failed\n"); return 4; }
    f = fopen(argv[1], "rb");
    if (f == NULL) { fprintf(stderr, "cannot open %s\n", argv[1]); return 4; }
    while ((byte = fgetc(f)) != EOF) {
        if (am_memory_storage_write8(&m->memory, address++, (uint8_t)byte) != AM_OK) {
            fprintf(stderr, "load failed\n"); fclose(f); return 4;
        }
    }
    fclose(f);
    vector_image[0] = (unsigned char)(BOOT_SSP >> 24);
    vector_image[1] = (unsigned char)((BOOT_SSP >> 16) & 0xFFu);
    vector_image[2] = (unsigned char)((BOOT_SSP >> 8) & 0xFFu);
    vector_image[3] = (unsigned char)(BOOT_SSP & 0xFFu);
    vector_image[4] = (unsigned char)(ENTRY_ADDRESS >> 24);
    vector_image[5] = (unsigned char)((ENTRY_ADDRESS >> 16) & 0xFFu);
    vector_image[6] = (unsigned char)((ENTRY_ADDRESS >> 8) & 0xFFu);
    vector_image[7] = (unsigned char)(ENTRY_ADDRESS & 0xFFu);
    if (am_memory_load_rom(&m->memory, vector_image, 8u) != AM_OK
            || am_machine_reset(m) != AM_OK
            || am_memory_set_overlay(&m->memory, 0) != AM_OK) {
        fprintf(stderr, "boot failed\n"); return 4;
    }
    last_vpos = m->timing.vpos;

    while (!m->cpu.stopped && steps < max_steps) {
        if (am_machine_step(m) != AM_OK) {
            fprintf(stderr, "step %llu failed\n", steps); return 2;
        }
        steps++;
        if (m->timing.vpos != last_vpos) {
            am_display_line_t l;
            last_vpos = m->timing.vpos;
            if (am_chipset_display_line(&m->chipset, &l) == AM_OK) {
                printf("L %llu %u %u %016llx\n", (unsigned long long)m->timing.cck,
                       (unsigned)l.vpos, (unsigned)l.units,
                       (unsigned long long)hash_line(&l));
                lines++;
            }
        }
        if (steps % SAMPLE_EVERY == 0ull) {
            uint16_t clx = 0u;
            (void)am_chipset_custom_read_effect(&m->chipset, AM_CHIPSET_CUSTOM_CLXDAT, &clx);
            printf("S %llu %llu %04x %016llx\n", steps, (unsigned long long)m->timing.cck,
                   (unsigned)clx, (unsigned long long)hash_state(&m->chipset));
            samples++;
        }
    }
    printf("END steps=%llu cck=%llu lines=%llu samples=%llu\n", steps,
           (unsigned long long)m->timing.cck, lines, samples);
#ifdef AM_RESEARCH_DENISE_DEFER_STATS
    {
        extern struct am_research_denise_stats {
            unsigned long long flushes, flush_write, flush_load_overflow, flush_clxdat, flush_line;
            unsigned long long clocks_replayed, loads_logged, quiet_runs, quiet_clocks;
            unsigned long long run_hist[9];
        } am_research_denise_stats;
        const struct am_research_denise_stats *st = &am_research_denise_stats;
        static const char *const k_b[9] = {"1","2-3","4-7","8-15","16-31","32-63","64-127","128+","loads-only"};
        int i;
        fprintf(stderr, "STATS flushes=%llu (write %llu, load-overflow %llu, clxdat %llu, line %llu) "
                "clocks_replayed=%llu loads_logged=%llu mean_run=%.1f\n",
                st->flushes, st->flush_write, st->flush_load_overflow, st->flush_clxdat, st->flush_line,
                st->clocks_replayed, st->loads_logged,
                st->flushes ? (double)st->clocks_replayed / (double)st->flushes : 0.0);
        for (i = 0; i < 9; i++) {
            fprintf(stderr, "STATS run %-10s %llu\n", k_b[i], st->run_hist[i]);
        }
        fprintf(stderr, "STATS quiet_runs=%llu quiet_clocks=%llu (%.1f%% of replayed clocks)\n",
                st->quiet_runs, st->quiet_clocks,
                st->clocks_replayed ? 100.0 * (double)st->quiet_clocks / (double)st->clocks_replayed : 0.0);
    }
#endif
    return 0;
}
