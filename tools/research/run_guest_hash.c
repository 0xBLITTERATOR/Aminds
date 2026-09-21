/*
 * run_guest_hash.c - RESEARCH ONLY (Roadmap §6). Not wired into CMake.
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
        fold(m.chipset.aud_percnt, sizeof m.chipset.aud_percnt);
        fold(m.chipset.aud_lencnt, sizeof m.chipset.aud_lencnt);
        fold(m.chipset.aud_state, sizeof m.chipset.aud_state);
        fold(m.chipset.aud_outsample, sizeof m.chipset.aud_outsample);
        fold(m.chipset.aud_datpend, sizeof m.chipset.aud_datpend);
        fold(m.chipset.aud_dr, sizeof m.chipset.aud_dr);
        fold(m.chipset.aud_dmasen, sizeof m.chipset.aud_dmasen);
        fold(m.chipset.aud_intreq2, sizeof m.chipset.aud_intreq2);
        fold(&m.chipset.aud_quiet, sizeof m.chipset.aud_quiet);
        fold(&m.chipset.intreq, sizeof m.chipset.intreq);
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
