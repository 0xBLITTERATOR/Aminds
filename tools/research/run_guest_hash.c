/*
 * run_guest_hash.c - RESEARCH ONLY (Roadmap §6). Not wired into CMake.
 *
 * R0484 extends the fold to DENISE: the six serializers and histories, the
 * shift count, the output latch, the hold, the two line buffers' units and the
 * line being built (colour, code and presence per period), CLXDAT and the
 * two quiet flags - so a change inside Denise is proved step-exact the way
 * R0481's change inside Paula was. The deferral (ADR-0054) is the same on
 * both sides of a compare, so folding the line being built at a step
 * boundary compares like with like.
 *
 * THE EQUIVALENCE PROOF for a behaviour-preserving optimisation. Boots the real
 * Kickstart with a given ADF and folds, AFTER EVERY MACHINE STEP, the audio
 * subsystem's whole observable state into an FNV-1a hash: the four period
 * counters, length counters, states, output samples, data-pending and request
 * flags, plus INTREQ, the CPU's PC and the colour clock. Two builds that print
 * the same hashes executed the same guest instructions at the same colour
 * clocks and held the same audio state at every one of them.
 *
 * It is stronger than a final-state compare: a divergence that later heals is
 * still caught, because every step contributes.
 *
 *   run_guest_hash <rom> <adf> <frames>
 */
#include <stdio.h>
#include <stdlib.h>
#include "aminds/am_machine.h"
#include "aminds/am_disk_medium.h"

static am_machine_t m;
static am_disk_medium_t med;
static uint8_t rom[262144];

static uint64_t h = 1469598103934665603ull;
static void fold(const void *p, size_t n)
{
    const unsigned char *b = (const unsigned char *)p;
    while (n--) { h ^= *b++; h *= 1099511628211ull; }
}

int main(int argc, char **argv)
{
    FILE *f; uint32_t frames, last = 0, next = 1000; uint64_t steps = 0;
    unsigned den_last_cur = 0u, den_last_units = 0u;

    if (argc < 4) return 2;
    f = fopen(argv[1], "rb"); if (!f) return 2;
    if (fread(rom, 1, sizeof rom, f) != sizeof rom) return 2; fclose(f);
    f = fopen(argv[2], "rb"); if (!f) return 2;
    if (fread(med.bytes, 1, sizeof med.bytes, f) != sizeof med.bytes) return 2; fclose(f);
    frames = (uint32_t)atol(argv[3]);

    if (am_machine_init(&m) != AM_OK) return 3;
    if (am_memory_load_rom(&m.memory, rom, (uint32_t)sizeof rom) != AM_OK) return 3;
    if (am_machine_reset(&m) != AM_OK) return 3;
    if (am_machine_disk_insert(&m, &med) != AM_OK) return 3;

    while (m.timing.frame < frames) {
        if (am_machine_step(&m) != AM_OK) return 4;
        steps++;
        {   /* R0559 (ADR-0041 Amendment A1 D5 O7): the exact counters, through the accessor (the stored field is not the model's value) */
            uint16_t pc[4]; unsigned q;
            for (q = 0u; q < 4u; q++) { pc[q] = am_chipset_aud_percnt(&m.chipset, q); }
            fold(pc, sizeof pc);
        }
        fold(m.chipset.aud_lencnt, sizeof m.chipset.aud_lencnt);
        fold(m.chipset.aud_state, sizeof m.chipset.aud_state);
        fold(m.chipset.aud_outsample, sizeof m.chipset.aud_outsample);
        fold(m.chipset.aud_datpend, sizeof m.chipset.aud_datpend);
        fold(m.chipset.aud_dr, sizeof m.chipset.aud_dr);
        fold(m.chipset.aud_dmasen, sizeof m.chipset.aud_dmasen);
        fold(m.chipset.aud_intreq2, sizeof m.chipset.aud_intreq2);
        fold(&m.chipset.aud_quiet, sizeof m.chipset.aud_quiet);
        fold(&m.chipset.intreq, sizeof m.chipset.intreq);
        fold(m.chipset.den_sr, sizeof m.chipset.den_sr);
        fold(m.chipset.den_hist, sizeof m.chipset.den_hist);
        fold(&m.chipset.den_sr_left, sizeof m.chipset.den_sr_left);
        fold(&m.chipset.den_out, sizeof m.chipset.den_out);
        fold(&m.chipset.den_hold, sizeof m.chipset.den_hold);
        fold(&m.chipset.den_units, sizeof m.chipset.den_units);
        fold(&m.chipset.den_done_units, sizeof m.chipset.den_done_units);
        fold(&m.chipset.den_pf_quiet, sizeof m.chipset.den_pf_quiet);
        fold(&m.chipset.den_spr_quiet, sizeof m.chipset.den_spr_quiet);
        fold(&m.chipset.clxdat, sizeof m.chipset.clxdat);
        /* The line buffers are folded INCREMENTALLY - only the periods emitted
         * since the previous step - so the fold is O(periods emitted) and not
         * O(periods x steps); every emitted period is still folded exactly once,
         * at the first step boundary after it exists. On a line change the tail
         * of the finished line is folded first, then the new line from 0. */
        {
            unsigned cur = m.chipset.den_cur, units = m.chipset.den_units;
            if (cur != den_last_cur) {
                unsigned done = m.chipset.den_done_units;
                if (done > den_last_units) {
                    fold(&m.chipset.den_line[cur ^ 1u][den_last_units], (size_t)(done - den_last_units) * sizeof m.chipset.den_line[0][0]);
                    fold(&m.chipset.den_code[cur ^ 1u][den_last_units], (size_t)(done - den_last_units));
                    fold(&m.chipset.den_spr[cur ^ 1u][den_last_units], (size_t)(done - den_last_units));
                }
                den_last_units = 0u; den_last_cur = cur;
            }
            if (units > den_last_units) {
                fold(&m.chipset.den_line[cur][den_last_units], (size_t)(units - den_last_units) * sizeof m.chipset.den_line[0][0]);
                fold(&m.chipset.den_code[cur][den_last_units], (size_t)(units - den_last_units));
                fold(&m.chipset.den_spr[cur][den_last_units], (size_t)(units - den_last_units));
                den_last_units = units;
            }
        }
        fold(&m.cpu.pc, sizeof m.cpu.pc);
        fold(&m.timing.cck, sizeof m.timing.cck);
        if (m.timing.frame != last) {
            last = m.timing.frame;
            if (last >= next) {
                printf("frame %5u  steps %10llu  hash %016llx\n", last,
                       (unsigned long long)steps, (unsigned long long)h);
                next += 1000;
            }
        }
    }
    printf("FINAL frame %u steps %llu cck %llu hash %016llx\n", m.timing.frame,
           (unsigned long long)steps, (unsigned long long)m.timing.cck,
           (unsigned long long)h);
    return 0;
}
