/*
 * run_guest_perf.c - RESEARCH ONLY (Roadmap §6). Not wired into CMake.
 *
 * Boots the real Kickstart with a given ADF on the HOST machine model and
 * prints, for every 250-frame window (5 s of Amiga time), how long the host
 * took - so the PHASES of a guest can be compared with the `ratio=` the board
 * printed for the same frames. The workload is deterministic: the same ROM,
 * ADF and frame count give the same guest instructions and colour clocks, so
 * two builds compared through this tool are compared AT IDENTICAL GUEST
 * WORKLOAD, which is the standing measurement rule.
 *
 * With -pg, glibc's moncontrol() restricts gprof sampling to a frame window.
 *
 * ROM and ADF are read in place; neither is copied or printed.
 *
 *   run_guest_perf <rom> <adf> <frames> [prof_from_frame prof_to_frame]
 */
#define _GNU_SOURCE
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <time.h>
#include "aminds/am_machine.h"
#include "aminds/am_disk_medium.h"

extern int moncontrol(int);
#pragma weak moncontrol

static am_machine_t m;
static am_disk_medium_t med;
static uint8_t rom[262144];

static double now_ms(void)
{
    struct timespec ts;
    clock_gettime(CLOCK_MONOTONIC, &ts);
    return (double)ts.tv_sec * 1000.0 + (double)ts.tv_nsec / 1e6;
}

int main(int argc, char **argv)
{
    FILE *f; size_t got;
    uint32_t frames, pf = 0, pt = 0, next = 250, last_frame = 0;
    uint64_t steps = 0, steps0 = 0, cck0 = 0;
    double t0;
    int prof_on = 0;

    if (argc < 4) { fprintf(stderr, "usage\n"); return 2; }
    f = fopen(argv[1], "rb"); if (!f) { perror("rom"); return 2; }
    got = fread(rom, 1, sizeof rom, f); fclose(f);
    if (got != sizeof rom) return 2;
    f = fopen(argv[2], "rb"); if (!f) { perror("adf"); return 2; }
    got = fread(med.bytes, 1, sizeof med.bytes, f); fclose(f);
    if (got != sizeof med.bytes) return 2;
    frames = (uint32_t)atol(argv[3]);
    if (argc >= 6) { pf = (uint32_t)atol(argv[4]); pt = (uint32_t)atol(argv[5]); }

    if (am_machine_init(&m) != AM_OK) return 3;
    if (am_memory_load_rom(&m.memory, rom, (uint32_t)sizeof rom) != AM_OK) return 3;
    if (am_machine_reset(&m) != AM_OK) return 3;
    if (am_machine_disk_insert(&m, &med) != AM_OK) return 3;
    if (moncontrol) moncontrol(0);

    t0 = now_ms();
    while (m.timing.frame < frames) {
        if (am_machine_step(&m) != AM_OK) { printf("step failed\n"); return 4; }
        steps++;
        if (m.timing.frame != last_frame) {
            last_frame = m.timing.frame;
            if (pt != 0 && moncontrol) {
                if (!prof_on && last_frame >= pf && last_frame < pt) { moncontrol(1); prof_on = 1; }
                if (prof_on && last_frame >= pt) { moncontrol(0); prof_on = 0; }
            }
            if (last_frame >= next) {
                double t1 = now_ms();
                printf("frames %5u-%5u  host_ms=%8.1f  steps=%8llu  cck/step=%5.1f  pc=$%08X bplcon0=$%04X dmacon=$%04X\n",
                       next - 250, next, t1 - t0,
                       (unsigned long long)(steps - steps0),
                       (double)(m.timing.cck - cck0) / (double)(steps - steps0),
                       m.cpu.pc, m.chipset.bplcon0, m.chipset.dmacon);
                t0 = t1; steps0 = steps; cck0 = m.timing.cck; next += 250;
            }
        }
    }
    return 0;
}
